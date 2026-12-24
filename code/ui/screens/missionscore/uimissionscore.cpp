/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/missionscore/uimissionscore.h"

#include "ui/rml/rmlsurface.h"
#include "ui/rml/rmlview.h"

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <utility>


// The emblem animation steps every 100 milliseconds in gamemd (0x6033f0).
static constexpr int EMBLEM_FRAME_MILLISECONDS = 100;


UIMissionScorePresenterClass::UIMissionScorePresenterClass(UIMissionScoreState const & state, UIClockClass & clock, std::function<bool(UIMapPreviewImage &)> next_picture) :
	State(state),
	Clock(clock),
	Next_Picture(std::move(next_picture))
{
	NextTime = Clock.Milliseconds();
	Refresh();
}


void UIMissionScorePresenterClass::Execute(UIIntent const & intent)
{
	// Escape does nothing, as on the original screen, so a player who skips the movie with it still sees the score.
	if (intent.Name == "continue" || intent.Name == "ok") {
		Choice = UIMissionScoreChoice::Continue;
	} else if (intent.Name == "replay") {
		Choice = UIMissionScoreChoice::Replay;
	} else if (intent.Name == "mainmenu") {
		Choice = UIMissionScoreChoice::MainMenu;
	} else {
		return;
	}
	Result = UI_RESULT_ACCEPTED;
}


void UIMissionScorePresenterClass::Refresh(void)
{
	int const now = Clock.Milliseconds();
	if (!HasEmblem || now < NextTime) {
		return;
	}
	NextTime = std::max(NextTime + EMBLEM_FRAME_MILLISECONDS, now);
	HasEmblem = Next_Picture && Next_Picture(Emblem);
	Emblem.Generation += HasEmblem;
}


namespace
{

class UIMissionScoreViewClass : public UIRmlViewClass
{
	public:
		explicit UIMissionScoreViewClass(UIMissionScorePresenterClass & presenter) :
			UIRmlViewClass(presenter, "missionscore.rml", "missionscore"),
			Data(presenter)
		{
		}

		virtual void Sync(void) override
		{
			Show_Surface("side-emblem", EmblemShown, Data.Emblem);
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			UIMissionScoreState & state = Data.State;
			return(model.Bind("title", &state.Title)
				&& model.Bind("mission", &state.Mission)
				&& model.Bind("rank", &state.Rank)
				&& model.Bind("message", &state.Message)
				&& model.Bind("enemieslabel", &state.EnemiesLabel)
				&& model.Bind("enemies", &state.EnemiesValue)
				&& model.Bind("parlabel", &state.ParLabel)
				&& model.Bind("par", &state.ParValue)
				&& model.Bind("yourlabel", &state.YourLabel)
				&& model.Bind("your", &state.YourValue)
				&& model.Bind("difficulty", &state.Difficulty)
				&& model.Bind("medal", &state.Medal)
				&& model.Bind("continuecaption", &state.ContinueCaption)
				&& model.Bind("continuetip", &state.ContinueTip));
		}

		virtual void Loaded(void) override
		{
			if (UIRmlSurfaceElementClass * emblem = rmlui_dynamic_cast<UIRmlSurfaceElementClass *>(Document()->GetElementById("side-emblem"))) {
				emblem->Set_Stretched(true);
			}
		}

	private:
		UIMissionScorePresenterClass & Data;
		int EmblemShown = 0;
};

}


std::unique_ptr<UIViewClass> UI_Mission_Score_View(UIMissionScorePresenterClass & presenter)
{
	return(std::make_unique<UIMissionScoreViewClass>(presenter));
}
