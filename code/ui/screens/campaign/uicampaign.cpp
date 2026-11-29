/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/campaign/uicampaign.h"

#include "campaignlistrules.h"
#include "ui/rml/rmlview.h"
#include "ui/uiclamp.h"

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>
#include <string>
#include <utility>


UICampaignPresenterClass::UICampaignPresenterClass(UICampaignState state) :
	State(std::move(state))
{
	Name_Difficulty();
	Name_Summary();
}


void UICampaignPresenterClass::Name_Difficulty(void)
{
	State.DifficultyName = UI_Name_At(State.DifficultyNames, State.Difficulty);
}


void UICampaignPresenterClass::Name_Summary(void)
{
	State.SummaryText = Index_In_Range(State.Selected, State.Entries.size()) ? State.Entries[State.Selected].Summary : std::string();
}


void UICampaignPresenterClass::Execute(UIIntent const & intent)
{
	if (intent.Name == "select") {
		if (Index_In_Range(intent.Value, State.Entries.size())) {
			State.Selected = intent.Value;
			Name_Summary();
		}
	} else if (intent.Name == "difficulty") {
		State.Difficulty = intent.Value;
		Name_Difficulty();
	} else if (intent.Name == "ok") {
		if (Index_In_Range(State.Selected, State.Entries.size())) {
			Picked = State.Entries[State.Selected];
		}
		Result = UI_RESULT_ACCEPTED;
	} else if (intent.Name == "missions") {
		MissionSelectRequested = true;
		Result = UI_RESULT_ACCEPTED;
	} else if (intent.Name == "cancel") {
		Result = UI_RESULT_CANCELLED;
	}
}


void UICampaignPresenterClass::Refresh(void)
{
}


namespace
{

class UICampaignViewClass : public UIRmlViewClass
{
	public:
		explicit UICampaignViewClass(UICampaignPresenterClass & presenter) :
			UIRmlViewClass(presenter, "campaign.rml", "campaign"),
			Data(presenter)
		{
		}

		virtual void Loaded(void) override
		{
			Rml::Element * dialog = Document()->GetElementById("reveal");
			if (dialog == nullptr) {
				return;
			}

			int const height = CampaignListRules::Dialog_Height(Data.State.ListHeight, Data.State.HasSummary);
			Rml::Element * list = Document()->GetElementById("campaigns");
			if (list != nullptr && Data.State.ListHeight != CampaignListRules::STOCK_LIST_HEIGHT) {
				list->SetProperty("height", std::to_string(Data.State.ListHeight) + "dp");
			}
			if (height != CampaignListRules::STOCK_DIALOG_HEIGHT) {
				dialog->SetProperty("height", std::to_string(height) + "dp");
				dialog->SetProperty("margin-top", std::to_string(-(height / 2)) + "dp");
			}

			if (Data.State.Top < 0) {
				return;
			}

			dialog->SetProperty("top", std::to_string(Data.State.Top) + "dp");
			dialog->SetProperty("margin-top", "0dp");
		}

		virtual void Sync(void) override
		{
			Model.DirtyVariable("selected");
			Model.DirtyVariable("summary");
			Model.DirtyVariable("difficulty");
			Model.DirtyVariable("difficultyname");
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UICampaignEntry> entry = model.RegisterStruct<UICampaignEntry>();
			if (!entry) {
				return(false);
			}
			entry.RegisterMember("description", &UICampaignEntry::Description);
			entry.RegisterMember("summary", &UICampaignEntry::Summary);
			entry.RegisterMember("campaign", &UICampaignEntry::Campaign);

			UICampaignState & state = Data.State;
			return(model.RegisterArray<std::vector<UICampaignEntry>>()
				&& model.Bind("entries", &state.Entries)
				&& model.Bind("selected", &state.Selected)
				&& model.Bind("difficulty", &state.Difficulty)
				&& model.Bind("difficultyname", &state.DifficultyName)
				&& model.Bind("summary", &state.SummaryText)
				&& model.Bind("hassummary", &state.HasSummary));
		}

	private:
		UICampaignPresenterClass & Data;
};

}


std::unique_ptr<UIViewClass> UI_Campaign_View(UICampaignPresenterClass & presenter)
{
	return(std::make_unique<UICampaignViewClass>(presenter));
}
