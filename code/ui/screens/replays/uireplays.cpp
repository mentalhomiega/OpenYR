/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/replays/uireplays.h"

#include "ui/rml/rmlview.h"
#include "ui/uiclamp.h"

#include <utility>


UIReplaysPresenterClass::UIReplaysPresenterClass(UIReplaysState state) :
	State(std::move(state))
{
}


/// <summary>
/// Carries out a request from the screen. Picking a row selects it. Play, Delete and a double-click
/// close the screen with the row selected; a screen with no rows has nothing to play or delete.
/// </summary>
void UIReplaysPresenterClass::Execute(UIIntent const & intent)
{
	bool const picked = Index_In_Range(State.Selected, State.Rows.size());

	if (intent.Name == "select") {
		if (Index_In_Range(intent.Value, State.Rows.size())) {
			State.Selected = intent.Value;
		}
	} else if (intent.Name == "open" || intent.Name == "play" || intent.Name == "ok") {
		if (picked) {
			Choice = UI_REPLAYS_PLAY;
			Result = UI_RESULT_ACCEPTED;
		}
	} else if (intent.Name == "delete") {
		if (picked) {
			Choice = UI_REPLAYS_DELETE;
			Result = UI_RESULT_ACCEPTED;
		}
	} else if (intent.Name == "keep") {
		if (picked) {
			Choice = UI_REPLAYS_KEEP;
			Result = UI_RESULT_ACCEPTED;
		}
	} else if (intent.Name == "record") {
		State.Record = (intent.Value != 0);
		if (Set_Record) {
			Set_Record(State.Record);
		}
	} else if (intent.Name == "cancel") {
		Result = UI_RESULT_CANCELLED;
	}
}


void UIReplaysPresenterClass::Refresh(void)
{
}


std::string UIReplaysPresenterClass::Status(void) const
{
	if (State.Selected < 0 || State.Selected >= (int)State.Rows.size()) {
		return(!State.Rows.empty() ? std::string() : State.Record ? State.EmptyText : State.OffText);
	}
	UIReplayRow const & row = State.Rows[(std::size_t)State.Selected];
	return(row.Fault.empty() ? row.Note : row.Fault);
}


bool UIReplaysPresenterClass::Is_Faulty(void) const
{
	return(Index_In_Range(State.Selected, State.Rows.size()) && !State.Rows[(std::size_t)State.Selected].Fault.empty());
}


std::string UIReplaysPresenterClass::Keep_Caption(void) const
{
	bool const kept = Index_In_Range(State.Selected, State.Rows.size()) && State.Rows[(std::size_t)State.Selected].Kept;
	return(kept ? State.UnkeepCaption : State.KeepCaption);
}


namespace
{

class UIReplaysViewClass : public UIRmlViewClass
{
	public:
		explicit UIReplaysViewClass(UIReplaysPresenterClass & presenter) :
			UIRmlViewClass(presenter, "replays.rml", "replays"),
			Data(presenter)
		{
		}

		virtual void Sync(void) override
		{
			Status = Data.Status();
			Faulty = Data.Is_Faulty();
			KeepCaption = Data.Keep_Caption();
			Model.DirtyVariable("faulty");
			Model.DirtyVariable("selected");
			Model.DirtyVariable("status");
			Model.DirtyVariable("keepcaption");
			Model.DirtyVariable("record");
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIReplayRow> row = model.RegisterStruct<UIReplayRow>();
			if (!row) {
				return(false);
			}
			row.RegisterMember("map", &UIReplayRow::Map);
			row.RegisterMember("players", &UIReplayRow::Players);
			row.RegisterMember("date", &UIReplayRow::Date);
			row.RegisterMember("length", &UIReplayRow::Length);
			row.RegisterMember("result", &UIReplayRow::Result);
			row.RegisterMember("fault", &UIReplayRow::Fault);

			Status = Data.Status();
			Faulty = Data.Is_Faulty();
			KeepCaption = Data.Keep_Caption();
			UIReplaysState & state = Data.State;
			return(model.RegisterArray<std::vector<UIReplayRow>>()
				&& model.Bind("rows", &state.Rows)
				&& model.Bind("selected", &state.Selected)
				&& model.Bind("title", &state.Title)
				&& model.Bind("playcaption", &state.PlayCaption)
				&& model.Bind("deletecaption", &state.DeleteCaption)
				&& model.Bind("backcaption", &state.BackCaption)
				&& model.Bind("keepcaption", &KeepCaption)
				&& model.Bind("faulty", &Faulty)
				&& model.Bind("record", &state.Record)
				&& model.Bind("status", &Status));
		}

	private:
		UIReplaysPresenterClass & Data;
		std::string Status;
		std::string KeepCaption;
		bool Faulty = false;
};

}


std::unique_ptr<UIViewClass> UI_Replays_View(UIReplaysPresenterClass & presenter)
{
	return(std::make_unique<UIReplaysViewClass>(presenter));
}
