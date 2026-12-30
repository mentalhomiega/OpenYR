/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// What the spectator interface shows of each player (docs/INGAME_UI.md, "Spectator view"). The figures the game does not keep
// are counted here from the calls below, only on a machine that watches, and are neither saved nor read by the simulation.

#pragma once

#include "houseset.h"
#include "watchtable.h"

#include <any>
#include <string>
#include <vector>

class HouseClass;
class TechnoClass;
class TechnoTypeClass;


struct WatchPlayer
{
	HouseClass * House = nullptr;
	std::string Name;
	std::string Flag;		// The picture file of the country's flag, or empty.
	WatchRGB Color;
	bool Defeated = false;
	WatchFigures Figures;
};

// The players of the match in house order, brought up to date by Watch_Stats_Update. Empty for a person who plays.
std::vector<WatchPlayer> const & Watch_Players(void);

// Reads the players' figures again, a few times a second, or at once with now. Called before each interface pass.
void Watch_Stats_Update(bool now = false);

// Forgets every figure, before the houses are deleted.
void Watch_Stats_Reset(void);

// The counts behind the figures, which a saved game does not hold, and putting them back.
std::any Watch_Stats_Copy(void);
void Watch_Stats_Put_Back(std::any const & counts);

// The match clock in seconds. It follows the frames in a skirmish and in a replay, so a replay played fast or paused shows the
// time of the match, and the time played in a network game.
int Watch_Clock_Seconds(void);

// The game reports ore delivered, other money earned, a loss with its killer (either may be NULL), and an executed event.
void Watch_Note_Harvest(HouseClass const * house, int credits);
void Watch_Note_Income(HouseClass const * house, int credits);
void Watch_Note_Kill(HouseClass const * killer, TechnoClass const & victim);
void Watch_Note_Loss(TechnoClass const & victim);
void Watch_Note_Event(int house, int type);

// The number of camera moves a player's machine reported. A number no machine sends is ignored.
void Watch_Note_Camera(int house, int moves);


// The value of the objects a watcher has selected, for each owner in house order.
struct WatchSelectedValue
{
	std::string Name;
	WatchRGB Color;
	int Count = 0;
	int Value = 0;

	bool operator==(WatchSelectedValue const & other) const {return(Name == other.Name && Count == other.Count && Value == other.Value);}
};
std::vector<WatchSelectedValue> Watch_Selected_Values(void);

// The object the card names. An empty name means nothing is selected.
struct WatchCard
{
	std::string Name;
	std::string Kind;
	std::string Owner;
	std::string Icon;
	std::string Cost;
	std::string Health;

	bool operator==(WatchCard const &) const = default;
};
WatchCard Watch_Selected_Card(void);

// The picture name a document gives to show a cameo: a type's name, or a superweapon type's name followed by
// WATCH_POWER_SUFFIX, and then WATCH_CAMEO_SUFFIX (uihudwatch.cpp makes the picture).
constexpr char const * WATCH_CAMEO_SUFFIX = ".cameo";
constexpr char const * WATCH_POWER_SUFFIX = ".power";
