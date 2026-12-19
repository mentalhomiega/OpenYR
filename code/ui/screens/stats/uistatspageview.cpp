/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/stats/uistatspage.h"

#include "ui/rml/rmlview.h"


namespace
{

class UIStatsPageViewClass : public UIRmlViewClass
{
	public:
		explicit UIStatsPageViewClass(UIStatsPagePresenterClass & presenter) :
			UIRmlViewClass(presenter, "stats.rml", "stats"),
			Data(presenter)
		{
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIStatsKindRow> kind = model.RegisterStruct<UIStatsKindRow>();
			Rml::StructHandle<UIStatsFactRow> fact = model.RegisterStruct<UIStatsFactRow>();
			Rml::StructHandle<UIStatsRecentRow> recent = model.RegisterStruct<UIStatsRecentRow>();
			if (!kind || !fact || !recent) {
				return(false);
			}
			kind.RegisterMember("label", &UIStatsKindRow::Label);
			kind.RegisterMember("played", &UIStatsKindRow::Played);
			kind.RegisterMember("won", &UIStatsKindRow::Won);
			kind.RegisterMember("lost", &UIStatsKindRow::Lost);
			kind.RegisterMember("left", &UIStatsKindRow::Left);
			kind.RegisterMember("time", &UIStatsKindRow::Time);
			fact.RegisterMember("label", &UIStatsFactRow::Label);
			fact.RegisterMember("value", &UIStatsFactRow::Value);
			recent.RegisterMember("date", &UIStatsRecentRow::Date);
			recent.RegisterMember("mode", &UIStatsRecentRow::Mode);
			recent.RegisterMember("map", &UIStatsRecentRow::Map);
			recent.RegisterMember("result", &UIStatsRecentRow::Result);
			recent.RegisterMember("score", &UIStatsRecentRow::Score);

			UIStatsPageState & state = Data.State;
			return(model.RegisterArray<std::vector<UIStatsKindRow>>()
				&& model.RegisterArray<std::vector<UIStatsFactRow>>()
				&& model.RegisterArray<std::vector<UIStatsRecentRow>>()
				&& model.Bind("kinds", &state.Kinds)
				&& model.Bind("facts", &state.Facts)
				&& model.Bind("recent", &state.Recent)
				&& model.Bind("title", &state.Title)
				&& model.Bind("scope", &state.Scope)
				&& model.Bind("notice", &state.Notice)
				&& model.Bind("empty", &state.Empty)
				&& model.Bind("hasmatches", &state.HasMatches)
				&& model.Bind("kindheading", &state.KindHeading)
				&& model.Bind("playedheading", &state.PlayedHeading)
				&& model.Bind("wonheading", &state.WonHeading)
				&& model.Bind("lostheading", &state.LostHeading)
				&& model.Bind("leftheading", &state.LeftHeading)
				&& model.Bind("timeheading", &state.TimeHeading)
				&& model.Bind("recentheading", &state.RecentHeading)
				&& model.Bind("dateheading", &state.DateHeading)
				&& model.Bind("mapheading", &state.MapHeading)
				&& model.Bind("resultheading", &state.ResultHeading)
				&& model.Bind("scoreheading", &state.ScoreHeading)
				&& model.Bind("resetcaption", &state.ResetCaption)
				&& model.Bind("backcaption", &state.BackCaption));
		}

	private:
		UIStatsPagePresenterClass & Data;
};

}


std::unique_ptr<UIViewClass> UI_Stats_Page_View(UIStatsPagePresenterClass & presenter)
{
	return(std::make_unique<UIStatsPageViewClass>(presenter));
}
