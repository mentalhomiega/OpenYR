/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/score/uiscore.h"

#include "ui/rml/rmlview.h"

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <utility>


// How long the figures take to count up.
static constexpr int COUNT_MILLISECONDS = 1200;

// score.rcss draws shorter rows past ROOMY_ROWS players, and scrolls the table past MOST_ROWS.
static constexpr int ROOMY_ROWS = 8;
static constexpr int MOST_ROWS = 16;


UIScorePresenterClass::UIScorePresenterClass(UIScoreState const & state, UIClockClass & clock, std::function<void(void)> report) :
	State(state),
	Clock(clock),
	Report(std::move(report))
{
	Show_Share(0.0);
}


void UIScorePresenterClass::Execute(UIIntent const & intent)
{
	// Enter and Escape go on, as the button does.
	if (intent.Name == "continue" || intent.Name == "ok" || intent.Name == "cancel") {
		Result = UI_RESULT_ACCEPTED;
	} else if (intent.Name == "report" && Report) {
		Report();
	}
}


void UIScorePresenterClass::Refresh(void)
{
	if (IsCounted) {
		return;
	}
	int const now = Clock.Milliseconds();
	if (Started < 0) {
		Started = now;
	}
	double const share = std::clamp((double)(now - Started) / COUNT_MILLISECONDS, 0.0, 1.0);
	Show_Share(share);
	IsCounted = share >= 1.0;
}


void UIScorePresenterClass::Show_Share(double share)
{
	int best = 1;
	for (UIScorePlayer const & player : State.Players) {
		best = std::max(best, player.Score);
	}
	for (UIScorePlayer & player : State.Players) {
		player.KillsShown = (int)(player.Kills * share);
		player.LossesShown = (int)(player.Losses * share);
		player.BuiltShown = (int)(player.Built * share);
		player.ScoreShown = (int)(player.Score * share);
		player.BarStyle = "width: " + std::to_string(std::max(0, player.ScoreShown) * 100.0 / best) + "%";
	}
}


namespace
{

class UIScoreViewClass : public UIRmlViewClass
{
	public:
		explicit UIScoreViewClass(UIScorePresenterClass & presenter) :
			UIRmlViewClass(presenter, "score.rml", "score"),
			Data(presenter)
		{
		}

		virtual void Sync(void) override
		{
			if (!Final) {
				Model.DirtyVariable("players");
				Final = Data.Counted();
			}
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIScorePlayer> player = model.RegisterStruct<UIScorePlayer>();
			if (!player) {
				return(false);
			}
			player.RegisterMember("rank", &UIScorePlayer::Rank);
			player.RegisterMember("name", &UIScorePlayer::Name);
			player.RegisterMember("country", &UIScorePlayer::Country);
			player.RegisterMember("outcome", &UIScorePlayer::Outcome);
			player.RegisterMember("chip", &UIScorePlayer::ChipStyle);
			player.RegisterMember("local", &UIScorePlayer::Local);
			player.RegisterMember("winner", &UIScorePlayer::Winner);
			player.RegisterMember("kills", &UIScorePlayer::KillsShown);
			player.RegisterMember("losses", &UIScorePlayer::LossesShown);
			player.RegisterMember("built", &UIScorePlayer::BuiltShown);
			player.RegisterMember("score", &UIScorePlayer::ScoreShown);
			player.RegisterMember("bar", &UIScorePlayer::BarStyle);

			UIScoreState & state = Data.State;
			return(model.RegisterArray<std::vector<UIScorePlayer>>()
				&& model.Bind("result", &state.Result)
				&& model.Bind("title", &state.Title)
				&& model.Bind("map", &state.Map)
				&& model.Bind("game", &state.Game)
				&& model.Bind("time", &state.Time)
				&& model.Bind("headplayer", &state.PlayerHeading)
				&& model.Bind("headkills", &state.KillsHeading)
				&& model.Bind("headlosses", &state.LossesHeading)
				&& model.Bind("headbuilt", &state.BuiltHeading)
				&& model.Bind("headscore", &state.ScoreHeading)
				&& model.Bind("continuecaption", &state.ContinueCaption)
				&& model.Bind("watching", &state.Watching)
				&& model.Bind("players", &state.Players));
		}

		virtual void Loaded(void) override
		{
			int const rows = (int)Data.State.Players.size();
			Document()->SetClass("rows-" + std::to_string(std::clamp(rows, 1, MOST_ROWS)), true);
			Document()->SetClass("compact", rows > ROOMY_ROWS);
			Document()->SetClass("scrolled", rows > MOST_ROWS);
		}

	private:
		UIScorePresenterClass & Data;
		bool Final = false;
};

}


std::unique_ptr<UIViewClass> UI_Score_View(UIScorePresenterClass & presenter)
{
	return(std::make_unique<UIScoreViewClass>(presenter));
}
