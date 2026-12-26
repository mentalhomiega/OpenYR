/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/players/uiplayers.h"

#include "ui/rml/rmlview.h"

#include <RmlUi/Core/ElementDocument.h>

#include <algorithm>
#include <chrono>
#include <utility>


namespace
{

// The most rows of the low window, and the most that stand at full height. A match keeps its number of houses, so the window keeps its size.
constexpr std::size_t FEW_ROWS = 4;
constexpr std::size_t ROOMY_ROWS = 8;


struct ActionWords
{
	char const * Caption;
	char const * Tip;
};


ActionWords Action_Words(UIPlayerRelation relation)
{
	switch (relation) {
		case UIPlayerRelation::Ally:	return { "Break", "Ends the alliance for both players" };
		case UIPlayerRelation::Offered:	return { "Withdraw", "Takes back the offer of an alliance" };
		case UIPlayerRelation::Asking:	return { "Accept", "Accepts the offer and forms the alliance" };
		default:						return { "Offer", "Offers an alliance, which forms when the other player accepts" };
	}
}


std::string Relation_Words(UIPlayerSeat const & seat, bool watching)
{
	if (watching) {
		return(seat.Team > 0 ? "Team " + std::to_string(seat.Team) : std::string("-"));
	}
	switch (seat.Relation) {
		case UIPlayerRelation::Self:	return("You");
		case UIPlayerRelation::Ally:	return("Ally");
		case UIPlayerRelation::Offered:	return("Ally offered");
		case UIPlayerRelation::Asking:	return("Offers alliance");
		case UIPlayerRelation::Enemy:	return("Enemy");
		default:						return("-");
	}
}


std::string State_Words(UIPlayerState state)
{
	switch (state) {
		case UIPlayerState::Defeated:	return("Defeated");
		case UIPlayerState::Left:		return("Left");
		case UIPlayerState::Observer:	return("Observer");
		default:						return("Playing");
	}
}

}


/// <summary>
/// Puts a seat into the words of the window.
/// </summary>
/// <param name="watching">The local player watches the match, so the row tells the team.</param>
UIPlayersRow UI_Players_Row(UIPlayerSeat const & seat, bool watching)
{
	UIPlayersRow row;
	row.House = seat.House;
	row.Name = seat.Name;
	row.Color = seat.Color;
	row.ChipStyle = seat.ChipStyle;
	row.Country = seat.State == UIPlayerState::Observer ? "-" : seat.Country.empty() ? "Unknown" : seat.Country;
	row.Relation = Relation_Words(seat, watching);
	row.State = State_Words(seat.State);
	row.Self = seat.Relation == UIPlayerRelation::Self;
	row.Out = seat.State != UIPlayerState::Playing;
	if (seat.State == UIPlayerState::Left && seat.Computer) {
		row.StateTip = "A computer plays on for this player";
	}

	if (seat.CanChange) {
		ActionWords const words = Action_Words(seat.Relation);
		row.Action = words.Caption;
		row.ActionTip = words.Tip;
		if (seat.LastEnemy) {
			row.ActionTip = "Not possible with the last enemy";
		}
		row.Disabled = seat.LastEnemy || seat.Pending;
	}
	return(row);
}


UIPlayersPresenterClass::UIPlayersPresenterClass(UIPlayersServiceClass & service) :
	Service(service)
{
	Refresh();
}


void UIPlayersPresenterClass::Execute(UIIntent const & intent)
{
	if (intent.Name == "alliance") {
		auto const row = std::find_if(Rows.begin(), Rows.end(), [&intent](UIPlayersRow const & each) { return(each.House == intent.Value); });
		if (row != Rows.end() && !row->Action.empty() && !row->Disabled) {
			Service.Toggle_Alliance(intent.Value);
			Refresh();
		}
	} else if (intent.Name == "removespectator") {
		// A row that has just moved under the pointer is not the one the press was meant for.
		if (std::chrono::steady_clock::now() - SpectatorsChanged >= SETTLE_TIME
			&& std::any_of(State.Spectators.begin(), State.Spectators.end(), [&intent](UISpectator const & each) { return(each.ID == intent.Value); })) {
			Service.Remove_Spectator(intent.Value);
			Refresh();
		}
	} else if (intent.Name == "close" || intent.Name == "ok" || intent.Name == "cancel") {
		Result = UI_RESULT_ACCEPTED;
	}
}


void UIPlayersPresenterClass::Refresh(void)
{
	std::vector<UISpectator> const before = std::move(State.Spectators);
	Service.Read(State);
	if (!Rows.empty() && State.Spectators != before) {
		SpectatorsChanged = std::chrono::steady_clock::now();
	}
	Rows.clear();
	for (UIPlayerSeat const & seat : State.Seats) {
		Rows.push_back(UI_Players_Row(seat, State.Watching));
	}
}


namespace
{

class UIPlayersViewClass : public UIRmlViewClass
{
	public:
		explicit UIPlayersViewClass(UIPlayersPresenterClass & presenter) :
			UIRmlViewClass(presenter, "players.rml", "players"),
			Data(presenter)
		{
		}

		// The rows change only when a house does, so the buttons keep the pointer and the focus.
		virtual void Sync(void) override
		{
			if (Data.Rows != Shown || Data.State.Alliances != Alliances) {
				Shown = Data.Rows;
				Alliances = Data.State.Alliances;
				Dirty({ "rows", "alliances" });
			}
			if (Data.State.Spectators != Spectators || Data.State.Served != Served) {
				Spectators = Data.State.Spectators;
				Served = Data.State.Served;
				Dirty({ "spectators", "served" });
			}
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIPlayersRow> row = model.RegisterStruct<UIPlayersRow>();
			if (!row) {
				return(false);
			}
			row.RegisterMember("house", &UIPlayersRow::House);
			row.RegisterMember("name", &UIPlayersRow::Name);
			row.RegisterMember("color", &UIPlayersRow::Color);
			row.RegisterMember("chip", &UIPlayersRow::ChipStyle);
			row.RegisterMember("country", &UIPlayersRow::Country);
			row.RegisterMember("relation", &UIPlayersRow::Relation);
			row.RegisterMember("state", &UIPlayersRow::State);
			row.RegisterMember("statetip", &UIPlayersRow::StateTip);
			row.RegisterMember("action", &UIPlayersRow::Action);
			row.RegisterMember("actiontip", &UIPlayersRow::ActionTip);
			row.RegisterMember("disabled", &UIPlayersRow::Disabled);
			row.RegisterMember("self", &UIPlayersRow::Self);
			row.RegisterMember("out", &UIPlayersRow::Out);

			Rml::StructHandle<UISpectator> spectator = model.RegisterStruct<UISpectator>();
			if (!spectator) {
				return(false);
			}
			spectator.RegisterMember("id", &UISpectator::ID);
			spectator.RegisterMember("name", &UISpectator::Name);
			spectator.RegisterMember("address", &UISpectator::Address);

			Shown = Data.Rows;
			Alliances = Data.State.Alliances;
			Spectators = Data.State.Spectators;
			Served = Data.State.Served;
			return(model.RegisterArray<std::vector<UIPlayersRow>>()
				&& model.RegisterArray<std::vector<UISpectator>>()
				&& model.Bind("spectators", &Spectators)
				&& model.Bind("served", &Served)
				&& model.Bind("rows", &Shown)
				&& model.Bind("watching", &Data.State.Watching)
				&& model.Bind("alliances", &Alliances));
		}

		virtual void Loaded(void) override
		{
			// Spectators come and go, so a window that lists them has its full height from the start.
			Document()->SetClass("served", Served);
			Document()->SetClass("few", Data.Rows.size() <= FEW_ROWS && !Served);
			Document()->SetClass("many", Data.Rows.size() > ROOMY_ROWS);
		}

	private:
		UIPlayersPresenterClass & Data;
		std::vector<UIPlayersRow> Shown;
		bool Alliances = false;
		std::vector<UISpectator> Spectators;
		bool Served = false;
};

}


std::unique_ptr<UIViewClass> UI_Players_View(UIPlayersPresenterClass & presenter)
{
	return(std::make_unique<UIPlayersViewClass>(presenter));
}
