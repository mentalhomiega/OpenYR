/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/missionlost/uimissionlost.h"

#include "ui/rml/rmlview.h"
#include "ui/uiclamp.h"

#include <utility>


UIMissionLostPresenterClass::UIMissionLostPresenterClass(UIMissionLostState state) :
	State(std::move(state))
{
	State.Saved = !State.SaveStamp.empty();
	Update_Caption();
}


void UIMissionLostPresenterClass::Execute(UIIntent const & intent)
{
	if (intent.Name == "load") {
		if (State.Saved) {
			Choice = UI_MISSION_LOST_LOAD;
			Result = UI_RESULT_ACCEPTED;
		}
	} else if (intent.Name == "restart") {
		Choice = UI_MISSION_LOST_RESTART;
		Result = UI_RESULT_ACCEPTED;
	} else if (intent.Name == "difficulty") {
		State.Difficulty = State.DifficultyNames.empty() ? 0 : (State.Difficulty + 1) % (int)State.DifficultyNames.size();
		Update_Caption();
	} else if (intent.Name == "menu") {
		Choice = UI_MISSION_LOST_MENU;
		Result = UI_RESULT_ACCEPTED;
	}
}


void UIMissionLostPresenterClass::Refresh(void)
{
}


void UIMissionLostPresenterClass::Update_Caption(void)
{
	State.DifficultyCaption = "Difficulty: " + (Index_In_Range(State.Difficulty, State.DifficultyNames.size())
		? State.DifficultyNames[State.Difficulty] : std::string());
}


namespace
{

class UIMissionLostViewClass : public UIRmlViewClass
{
	public:
		explicit UIMissionLostViewClass(UIMissionLostPresenterClass & presenter) :
			UIRmlViewClass(presenter, "missionlost.rml", "missionlost"),
			Data(presenter)
		{
		}

		virtual void Sync(void) override
		{
			Model.DirtyVariable("difficulty");
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			return(model.Bind("mission", &Data.State.Mission)
				&& model.Bind("stamp", &Data.State.SaveStamp)
				&& model.Bind("saved", &Data.State.Saved)
				&& model.Bind("difficulty", &Data.State.DifficultyCaption));
		}

	private:
		UIMissionLostPresenterClass & Data;
};

}


std::unique_ptr<UIViewClass> UI_Mission_Lost_View(UIMissionLostPresenterClass & presenter)
{
	return(std::make_unique<UIMissionLostViewClass>(presenter));
}
