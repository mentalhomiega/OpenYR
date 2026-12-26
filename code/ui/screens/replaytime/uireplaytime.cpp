/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/replaytime/uireplaytime.h"

#include "ui/rml/rmlview.h"

#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/Elements/ElementFormControlInput.h>

#include <utility>


UIReplayTimePresenterClass::UIReplayTimePresenterClass(std::function<std::string(void)> place, std::function<std::string(std::string const &)> go_to) :
	Place(std::move(place)),
	GoTo(std::move(go_to))
{
	Refresh();
}


void UIReplayTimePresenterClass::Execute(UIIntent const & intent)
{
	if (intent.Name == "cancel") {
		Result = UI_RESULT_CANCELLED;
		return;
	}
	if (intent.Name == "time") {
		if (State.Time != intent.Text) {
			State.Time = intent.Text;
			State.Fault.clear();
		}
		// The field queues a change with the line break when Enter is pressed in it.
		if (intent.Value == 0) {
			return;
		}
	} else if (intent.Name != "accept" && intent.Name != "ok") {
		return;
	}
	State.Fault = GoTo(State.Time);
	if (State.Fault.empty()) {
		Result = UI_RESULT_ACCEPTED;
	}
}


void UIReplayTimePresenterClass::Refresh(void)
{
	State.Place = Place();
}


namespace
{

class UIReplayTimeViewClass : public UIRmlViewClass
{
	public:
		explicit UIReplayTimeViewClass(UIReplayTimePresenterClass & presenter) :
			UIRmlViewClass(presenter, "replaytime.rml", "replaytime"),
			Data(presenter)
		{
		}

		virtual void Sync(void) override
		{
			if (Shown != Data.State) {
				Shown = Data.State;
				Dirty({"time", "place", "fault"});
			}
		}

		virtual void Placed(void) override
		{
			UIRmlViewClass::Placed();
			if (IsFocused) {
				return;
			}
			if (Rml::Element * const field = Document() != nullptr ? Document()->GetElementById("time") : nullptr) {
				IsFocused = field->Focus();
			}
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			return(model.Bind("time", &Data.State.Time) && model.Bind("place", &Data.State.Place) && model.Bind("fault", &Data.State.Fault));
		}

	private:
		UIReplayTimePresenterClass & Data;
		UIReplayTimeState Shown;
		bool IsFocused = false;
};

}


std::unique_ptr<UIViewClass> UI_Replay_Time_View(UIReplayTimePresenterClass & presenter)
{
	return(std::make_unique<UIReplayTimeViewClass>(presenter));
}
