/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "_ui.h"
#include "data.h"
#include "globals.h"
#include "house.h"
#include "houstype.h"
#include "ipxmgr.h"
#include "lobbycolor.h"
#include "playerdisplay.h"
#include "queue.h"
#include "replay.h"
#include "scenario.h"
#include "session.h"
#include "strutil.h"
#include "ui/screens/colorpick/uicolorpick.h"
#include "ui/screens/players/uiplayers.h"
#include "ui/uienginehost.h"
#include "ui/uiview.h"
#include "watchlive.h"
#include "watchview.h"

#include <algorithm>
#include <string>
#include <vector>


namespace
{

// How long a button stays locked when the change it asked for never comes.
constexpr int PENDING_FRAMES = TICKS_PER_SECOND * 5;


// The name the lobby gives the color a house plays in, which every player sees the same in any color view.
std::string Color_Word(HouseClass const & house)
{
	std::string stock;
	for (int index = 0; index < Match_Color_Count(); index++) {
		if (Session.Color_Index_To_Scheme(index) == house.Scheme) {
			stock = UI_Stock_Color_Label(index);
			break;
		}
	}
	return(UI_Color_Name(stock, house.CustomColor));
}


// Everyone sees a person's country on the loading screen. A computer's is known from the lobby, unless the lobby left it to chance.
bool Knows_Country(HouseClass const & house, bool person)
{
	// Someone who watches, a defeated player included, is given the whole map.
	bool const sees_all = Is_Watching_Match() || PlayerPtr->Is_Watching();
	if (person || sees_all || PlayerPtr->Is_Ally(&house)) {
		return(true);
	}
	for (int index = 0; index < Session.Computers.Count(); index++) {
		NodeNameType const & seat = *Session.Computers[index];
		if (seat.Player.ID == house.HeapID) {
			return(seat.Player.House >= 0 && !seat.Player.IsRandomHouse);
		}
	}
	return(false);
}


UIPlayerRelation Relation_To(HouseClass const & house, bool person)
{
	if (&house == PlayerPtr) {
		return(UIPlayerRelation::Self);
	}
	if (house.IsObserver) {
		return(UIPlayerRelation::None);
	}
	bool const ours = PlayerPtr->Is_Ally(&house);
	bool const theirs = house.Is_Ally(PlayerPtr);
	if (ours && theirs) {
		return(UIPlayerRelation::Ally);
	}
	if (ours) {
		return(UIPlayerRelation::Offered);
	}
	// The game announces an offer only when a person makes it.
	return(theirs && person ? UIPlayerRelation::Asking : UIPlayerRelation::Enemy);
}


UIPlayerState State_Of(HouseClass const & house, bool person)
{
	bool const network = Session.Type == GAME_IPX || Session.Type == GAME_INTERNET;
	if (network && house.IsHuman && &house != PlayerPtr && !Replay_Is_Playing() && Ipx.Connection_Index(house.HeapID) == ConnManClass::CONNECTION_NONE) {
		return(UIPlayerState::Left);
	}
	if (house.IsObserver) {
		return(UIPlayerState::Observer);
	}
	if (house.IsDefeated) {
		return(UIPlayerState::Defeated);
	}
	return(person && !house.IsHuman ? UIPlayerState::Left : UIPlayerState::Playing);
}


// Numbers the groups of houses that are allied with each other, in the order of the list.
void Number_Teams(std::vector<UIPlayerSeat> & seats)
{
	int teams = 0;
	for (UIPlayerSeat & seat : seats) {
		if (seat.Team != 0 || seat.State == UIPlayerState::Observer) {
			continue;
		}
		HouseClass const & house = *Houses[seat.House];
		for (UIPlayerSeat & other : seats) {
			HouseClass const & mate = *Houses[other.House];
			if (&other != &seat && other.Team == 0 && house.Is_Ally(&mate) && mate.Is_Ally(&house)) {
				if (seat.Team == 0) {
					seat.Team = ++teams;
				}
				other.Team = seat.Team;
			}
		}
	}
}


int List_Rank(UIPlayerSeat const & seat)
{
	return(seat.Relation == UIPlayerRelation::Self ? 0 : seat.State == UIPlayerState::Observer ? 2 : 1);
}


class UIPlayersEngineServiceClass : public UIPlayersServiceClass
{
	public:
		virtual void Read(UIPlayersState & state) override
		{
			state.Seats.clear();
			state.Watching = Is_Watching_Match();

			// The people of a match get the first houses and its computers the rest, and a house keeps its place when its player leaves.
			int seats = 0;
			for (int index = 0; index < Houses.Count(); index++) {
				seats += !Houses[index]->Class->IsMultiplayPassive;
			}
			int const people = seats - Session.Options.AIPlayers;

			int position = 0;
			for (int index = 0; index < Houses.Count(); index++) {
				HouseClass const & house = *Houses[index];
				if (!house.Class->IsMultiplayPassive) {
					state.Seats.push_back(Seat_Of(house, position++ < people, state.Watching));
				}
			}
			std::stable_sort(state.Seats.begin(), state.Seats.end(), [](UIPlayerSeat const & left, UIPlayerSeat const & right) {
				return(List_Rank(left) < List_Rank(right));
			});

			if (state.Watching) {
				Number_Teams(state.Seats);
			}
			state.Served = Watch_Live_Is_Serving();
			state.Spectators.clear();
			for (WatchStream::WatcherType const & who : Watch_Live_Spectators()) {
				state.Spectators.push_back(UISpectator{static_cast<int>(who.ID), who.Name, who.Address != 0 ? Address_Text(who.Address) : std::string()});
			}
			state.Alliances = std::any_of(state.Seats.begin(), state.Seats.end(), [](UIPlayerSeat const & seat) { return(seat.CanChange); });
		}

		virtual void Toggle_Alliance(int house) override
		{
			if (Queue_Alliance(Houses[house])) {
				PendingHouse = house;
				PendingAlly = !PlayerPtr->Is_Ally(Houses[house]);
				PendingUntil = Frame + PENDING_FRAMES;
			}
		}

		virtual void Remove_Spectator(int id) override
		{
			Watch_Live_Remove(static_cast<std::uint32_t>(id));
		}

	private:
		UIPlayerSeat Seat_Of(HouseClass const & house, bool person, bool watching)
		{
			UIPlayerSeat seat;
			seat.House = house.HeapID;
			seat.Name = Session.Shown_Name(&house);
			seat.Color = Color_Word(house);
			seat.ChipStyle = "background-color: " + UI_Color_CSS(House_Display_RGB(&house));
			seat.Computer = !house.IsHuman;
			if (Knows_Country(house, person)) {
				seat.Country = house.Class->Full_Name();
			}
			seat.Relation = Relation_To(house, person);
			seat.State = State_Of(house, person);
			seat.CanChange = !watching && seat.State == UIPlayerState::Playing && Alliance_Can_Change(&house);
			seat.LastEnemy = seat.CanChange && !PlayerPtr->Is_Ally(&house) && !PlayerPtr->Is_Allowed_To_Ally(&house);
			seat.Pending = seat.House == PendingHouse && PlayerPtr->Is_Ally(&house) != PendingAlly && Frame < PendingUntil;
			return(seat);
		}

		int PendingHouse = -1;
		bool PendingAlly = false;
		int PendingUntil = 0;
};

}


void UI_Players_Dialog(void)
{
	UIPlayersEngineServiceClass service;
	UIPlayersPresenterClass presenter(service);
	std::unique_ptr<UIViewClass> view = UI_Players_View(presenter);
	UI_Run_Modal(*view);
}
