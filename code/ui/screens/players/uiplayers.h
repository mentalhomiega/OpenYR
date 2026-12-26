/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/uiscreen.h"

#include <chrono>
#include <memory>
#include <string>
#include <vector>

class UIViewClass;


enum class UIPlayerRelation
{
	Self,
	Enemy,
	Ally,
	Offered,	// The local player offered an alliance that is not answered.
	Asking,		// The player offered one to the local player.
	None,		// Nothing to tell: an observer.
};


enum class UIPlayerState
{
	Playing,
	Defeated,
	Left,
	Observer,
};


// One house of the match, as the local player may know it.
struct UIPlayerSeat
{
	int House = -1;
	std::string Name;
	std::string Color;
	std::string ChipStyle;
	// Empty while the local player cannot know it.
	std::string Country;
	bool Computer = false;
	UIPlayerRelation Relation = UIPlayerRelation::Enemy;
	UIPlayerState State = UIPlayerState::Playing;
	// The number of its team, for someone who watches the match, or zero.
	int Team = 0;
	// The alliance with this house is the local player's to change.
	bool CanChange = false;
	// An alliance now would leave the local player no enemy.
	bool LastEnemy = false;
	// A change is on its way to every machine.
	bool Pending = false;
};


// Somebody who watches the match late, as its host knows them.
struct UISpectator
{
	int ID = 0;
	std::string Name;
	std::string Address;

	bool operator==(UISpectator const &) const = default;
};


struct UIPlayersState
{
	std::vector<UIPlayerSeat> Seats;
	// This machine serves the match to late spectators, so the window lists them.
	bool Served = false;
	std::vector<UISpectator> Spectators;
	// The local player watches the match, so the list shows teams in place of relations.
	bool Watching = false;
	// Alliances can be changed in this match.
	bool Alliances = false;
};


class UIPlayersServiceClass
{
	public:
		virtual ~UIPlayersServiceClass(void) = default;
		virtual void Read(UIPlayersState & state) = 0;
		// Asks every machine to offer, accept, take back or break the alliance with a house.
		virtual void Toggle_Alliance(int house) = 0;
		// Ends the view of a late spectator for the rest of the match.
		virtual void Remove_Spectator(int id) = 0;
};


// A seat in the words the window shows.
struct UIPlayersRow
{
	int House = -1;
	std::string Name;
	std::string Color;
	std::string ChipStyle;
	std::string Country;
	std::string Relation;
	std::string State;
	std::string StateTip;
	// The caption of the alliance button, or empty for a row without one.
	std::string Action;
	std::string ActionTip;
	bool Disabled = false;
	bool Self = false;
	bool Out = false;

	bool operator==(UIPlayersRow const &) const = default;
};


UIPlayersRow UI_Players_Row(UIPlayerSeat const & seat, bool watching);


class UIPlayersPresenterClass : public UIPresenterClass
{
	public:
		explicit UIPlayersPresenterClass(UIPlayersServiceClass & service);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		UIPlayersState State;
		std::vector<UIPlayersRow> Rows;

	private:
		// How long the Remove buttons stay idle after the list of spectators changed.
		static constexpr std::chrono::milliseconds SETTLE_TIME{600};

		UIPlayersServiceClass & Service;
		std::chrono::steady_clock::time_point SpectatorsChanged;
};


std::unique_ptr<UIViewClass> UI_Players_View(UIPlayersPresenterClass & presenter);

// Lists the houses of the match until the player closes the window. A network match goes on under it.
void UI_Players_Dialog(void);
