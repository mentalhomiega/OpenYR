/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/uipreview.h"
#include "ui/uiscreen.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

class UIViewClass;


enum UIScenarioChoice
{
	UI_SCENARIO_ACCEPT,
	UI_SCENARIO_CANCEL,
};


struct UIScenarioState;


class UIScenarioServiceClass
{
	public:
		virtual ~UIScenarioServiceClass(void) = default;
		virtual void Preview(int index, UIMapPreviewImage & image) = 0;
		virtual void Read(UIScenarioState & state) = 0;
		virtual int Random(void) = 0;
		/// Reads the start positions of some maps whose Players is UI_SCENARIO_PLAYERS_UNREAD, for a moment only, so that
		/// the screen stays live. Returns true when it has read the last of them.
		virtual bool Read_Players(UIScenarioState &) {return(false);}
		/// The player starred the map, or took its star away. Screens with no favourites keep this.
		virtual void Set_Favorite(std::string const &, bool) {}
		/// Opens the folder a downloaded map goes in.
		virtual void Open_Folder(void) {}
};


/// How the list orders the maps it shows.
enum UIScenarioOrder
{
	UI_SCENARIO_ORDER_NAME,
	UI_SCENARIO_ORDER_PLAYERS,
};


/// Which maps the list shows.
enum UIScenarioView
{
	UI_SCENARIO_VIEW_ALL,
	UI_SCENARIO_VIEW_FAVORITES,
	UI_SCENARIO_VIEW_RECENT,
};


/// The player count of a map whose file has not been read yet.
constexpr int UI_SCENARIO_PLAYERS_UNREAD = -1;


/// One map the engine offers. Players is the number of start positions, or 0 when the map could not be read.
struct UIScenarioEntry
{
	std::string Label;
	std::string File;
	int Players = 0;
	// False for a map the chosen game mode does not offer, which the list never shows.
	bool InMode = true;
	// Starred by the player, and its place among the last maps played (1 for the newest, 0 for none).
	bool Favorite = false;
	int Recent = 0;
};


/// One line of the list: a map that passes the search and the player count, in the chosen order.
/// Index is the map's place in UIScenarioState::Entries.
struct UIScenarioRow
{
	std::string Label;
	std::string Count;
	int Index = 0;
	bool Favorite = false;
};


struct UIScenarioState
{
	std::vector<UIScenarioEntry> Entries;
	std::vector<UIScenarioRow> Rows;
	// The player count filter. Value 0 stands for any number of players.
	std::vector<UIChoice> Counts;

	// The map highlighted, as a place in Entries.
	int Selected = 0;

	std::string Filter;
	int Players = 0;
	int Order = UI_SCENARIO_ORDER_NAME;

	// Whether the list shows stars and the choice of Favourites and Recent (a mod can turn them off),
	// and which of the views is chosen.
	bool FavoritesOn = false;
	int View = UI_SCENARIO_VIEW_ALL;
	// What the empty list says.
	std::string Nothing;
	// Whether the screen can make a random map.
	bool RandomOffered = true;
	// Whether only the listed maps can make a name need its file name beside it. The game ships a map again under one name
	// for each mode that needs its own copy.
	bool NamesInMode = false;

	// Text the screen shows: how many maps pass the filter, and the highlighted map's players and file.
	std::string Summary;
	std::string Detail;
	std::string File;

	// Changes whenever the rows or the texts do, so the view knows to redraw.
	unsigned Generation = 0;

	UIMapPreviewImage Preview;
};


class UIScenarioPresenterClass : public UIPresenterClass
{
	public:
		UIScenarioPresenterClass(UIScenarioServiceClass & service, UIScenarioState state);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;

		/// Rebuilds the rows, the player count choices and the texts from the entries, the search text,
		/// the player count and the order. A highlighted map the filter hides gives way to the first row.
		void Rebuild(void);

		UIScenarioState State;
		UIScenarioChoice Choice = UI_SCENARIO_CANCEL;

	private:
		void Select(int index);
		void Step(int rows);

		UIScenarioServiceClass & Service;
};


std::unique_ptr<UIViewClass> UI_Scenario_View(UIScenarioPresenterClass & presenter);

UIScenarioServiceClass & UI_Scenario_Service(void);
void UI_Scenario_State(UIScenarioState & state);

// The service, when there is one, runs as well while the screen is open, and closes it by returning true.
bool UI_Scenario_Dialog(std::function<bool(void)> const & service = nullptr);

// Limits the next dialogs to the maps a mode of Match_Lobby offers, by its place in the skirmish or the network lobby's
// list, and to a random map only when one of the game's own modes takes it; -1 lists every map.
void UI_Scenario_Dialog_Mode(bool network, int mode);

// Whether the next dialogs offer to make a random map and list the one made before; on until it is turned off.
void UI_Scenario_Dialog_Random(bool offered);
