/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks that a remembered skirmish setup comes back onto a map. The text of each row is read with
// UI_Skirmish_Slot_Parse and the presenter settles the rows, as the lobby does when it opens. A
// map with fewer start spots keeps only the rows it can seat, a side or start the lists no longer
// hold falls back to Random, and clashing colors or starts are resolved. Needs no game data.

#include "ui/screens/skirmish/uiskirmish.h"
#include "ui/uimappins.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace {

int Failures = 0;
int Checked = 0;

void Check(bool condition, char const * what)
{
	Checked++;
	if (!condition) {
		Failures++;
		std::printf("FAIL: %s\n", what);
	}
}


class NoServiceClass : public UISkirmishServiceClass
{
	public:
		virtual void Pick_Map(UISkirmishState &) override {}
		virtual bool Can_Start(UISkirmishState const &) override { return true; }
};


/// The lists the lobby builds: Random and three countries, eight colors, teams
/// None to four, and Random followed by one numbered start for each of the map's start spots.
UISkirmishState Lobby_State(int start_spots)
{
	UISkirmishState state;

	UISkirmishOption random;
	random.Label = "Random";
	random.Value = -1;
	state.Sides.push_back(random);
	for (int value = 10; value < 13; value++) {
		UISkirmishOption side;
		side.Label = "Country " + std::to_string(value);
		side.Value = value;
		state.Sides.push_back(side);
	}
	UISkirmishOption watch;
	watch.Label = "Spectator";
	watch.Value = -1000;
	watch.Watch = true;
	state.Sides.push_back(watch);

	for (int index = 0; index < 8; index++) {
		UISkirmishOption color;
		color.Label = "Color " + std::to_string(index);
		color.Value = index;
		state.Colors.push_back(color);
	}

	for (int index = 0; index <= UI_SKIRMISH_MAX_TEAMS; index++) {
		UISkirmishOption team;
		team.Label = std::to_string(index);
		team.Value = index;
		state.Teams.push_back(team);
	}

	UISkirmishOption start;
	start.Label = "Random";
	start.Value = 0;
	state.Starts.push_back(start);
	for (int index = 1; index <= start_spots; index++) {
		start.Label = std::to_string(index);
		start.Value = index;
		state.Starts.push_back(start);
	}

	state.Slots.assign(UI_SKIRMISH_MAX_SLOTS, UISkirmishSlot());
	for (int row = 0; row < UI_SKIRMISH_MAX_SLOTS; row++) {
		state.Slots[row].Kind = row == 1 ? UI_SKIRMISH_SLOT_MEDIUM : UI_SKIRMISH_SLOT_OPEN;
		state.Slots[row].Color = row;
	}
	return(state);
}


/// Reads the remembered rows onto a lobby for a map with the given start spots, as the lobby does.
UISkirmishPresenterClass Restore(int start_spots, char const * const (&texts)[UI_SKIRMISH_MAX_SLOTS])
{
	UISkirmishState state = Lobby_State(start_spots);
	for (int row = 0; row < UI_SKIRMISH_MAX_SLOTS; row++) {
		UI_Skirmish_Slot_Parse(state, row, texts[row] != nullptr ? texts[row] : "");
	}
	static NoServiceClass service;
	return(UISkirmishPresenterClass(service, std::move(state)));
}


char const * const FOUR_PLAYERS[UI_SKIRMISH_MAX_SLOTS] = {
	"0,-1,0,0,0,0,0,-1", "3,11,1,2,1,0,1,-1", "4,10,2,3,1,0,0,-1", "2,-1,3,4,2,0,2,1", "", "", "", "",
};

}


int main(void)
{
	// Every row comes back as it was saved, when the map has a start spot for each player.
	{
		UISkirmishPresenterClass presenter = Restore(4, FOUR_PLAYERS);
		Check(presenter.State.Rows == 4, "four rows on a four-start map");
		Check(presenter.State.Computer_Count() == 3, "three computers on a four-start map");
		for (int row = 0; row < 4; row++) {
			Check(UI_Skirmish_Slot_Text(presenter.State, row) == FOUR_PLAYERS[row], "saved row text comes back unchanged");
		}
	}

	// A map with fewer start spots than the saved players keeps the rows it can seat.
	{
		UISkirmishPresenterClass presenter = Restore(2, FOUR_PLAYERS);
		Check(presenter.State.Rows == 2, "two rows on a two-start map");
		Check(presenter.State.Computer_Count() == 1, "one computer on a two-start map");
		Check(presenter.State.Is_Active(1), "the first computer keeps its row");
		Check(!presenter.State.Is_Active(2), "a row past the map's start spots is not active");
		Check(!presenter.State.Slots[2].Shown && !presenter.State.Slots[3].Shown, "rows past the map's start spots are hidden");
		Check(UI_Skirmish_Slot_Text(presenter.State, 1) == FOUR_PLAYERS[1], "the kept row keeps its choices");
	}

	// A country the lists no longer hold becomes Random.
	{
		char const * texts[UI_SKIRMISH_MAX_SLOTS] = {"0,-1,0,0,0,0", "3,77,1,2,1,0", "", "", "", "", "", ""};
		UISkirmishPresenterClass presenter = Restore(4, texts);
		Check(UI_Skirmish_Slot_Text(presenter.State, 1) == "3,-1,1,2,1,0,0,-1", "a country that is gone becomes Random");
	}

	// A start the map does not have becomes Random.
	{
		char const * texts[UI_SKIRMISH_MAX_SLOTS] = {"0,-1,0,0,0,0", "3,11,1,9,1,0", "", "", "", "", "", ""};
		UISkirmishPresenterClass presenter = Restore(4, texts);
		Check(UI_Skirmish_Slot_Text(presenter.State, 1) == "3,11,1,0,1,0,0,-1", "a start the map lacks becomes Random");
	}

	// A kind outside the list is held at the last kind.
	{
		char const * texts[UI_SKIRMISH_MAX_SLOTS] = {"0,-1,0,0,0,0", "9,11,1,2,1,0", "", "", "", "", "", ""};
		UISkirmishPresenterClass presenter = Restore(4, texts);
		Check(presenter.State.Slots[1].Kind == UI_SKIRMISH_SLOT_KINDS - 1, "a kind past the list is held at the last kind");
	}

	// Two rows that saved the same color end with different colors.
	{
		char const * texts[UI_SKIRMISH_MAX_SLOTS] = {"0,-1,0,0,0,0", "3,11,1,2,1,0", "4,10,1,3,1,0", "", "", "", "", ""};
		UISkirmishPresenterClass presenter = Restore(4, texts);
		Check(presenter.State.Slots[1].Color != presenter.State.Slots[2].Color, "clashing colors are separated");
	}

	// Two rows that saved the same start keep it on the first row only.
	{
		char const * texts[UI_SKIRMISH_MAX_SLOTS] = {"0,-1,0,0,0,0", "3,11,1,2,1,0", "4,10,2,2,1,0", "", "", "", "", ""};
		UISkirmishPresenterClass presenter = Restore(4, texts);
		Check(presenter.State.Slots[1].Start == 2 && presenter.State.Slots[2].Start == 0, "a start two rows share goes to the first row only");
	}

	// A row with no saved text keeps the lobby's default.
	{
		char const * texts[UI_SKIRMISH_MAX_SLOTS] = {"0,-1,0,0,0,0", "", "", "", "", "", "", ""};
		UISkirmishPresenterClass presenter = Restore(4, texts);
		Check(presenter.State.Slots[1].Kind == UI_SKIRMISH_SLOT_MEDIUM, "a row with no saved text keeps the default computer");
		Check(presenter.State.Slots[2].Kind == UI_SKIRMISH_SLOT_OPEN, "a row with no saved text keeps the default open seat");
	}

	// A map that lists no start spots shows the default two rows.
	{
		UISkirmishPresenterClass presenter = Restore(0, FOUR_PLAYERS);
		Check(presenter.State.Rows == 2, "a map with no start spots shows the default rows");
	}

	// A setup keeps its count of added rows, so computers a smaller map hides do not come back as added rows.
	{
		char const * texts[UI_SKIRMISH_MAX_SLOTS] = {"0,-1,0,0,0,0", "3,11,1,2,1,0", "3,11,2,0,0,0", "", "", "", "", "3,11,7,0,0,0"};
		UISkirmishState state = Lobby_State(2);
		for (int row = 0; row < 8; row++) {
			UI_Skirmish_Slot_Parse(state, row, texts[row] != nullptr ? texts[row] : "");
		}
		Check(UI_Skirmish_Extra_Rows(state, 0) == 0, "a setup saved with no added rows gets none back");
		Check(UI_Skirmish_Extra_Rows(state, 2) == 2, "a setup saved with added rows gets them back");
		Check(UI_Skirmish_Extra_Rows(state, -1) == 6, "a setup saved without the count reaches its last computer");
	}

	// A person who watches takes no start or team, and the match needs two computer sides that can fight.
	{
		char const * const watching[UI_SKIRMISH_MAX_SLOTS] = {
			"0,-1000,0,2,1,0", "3,11,1,2,1,0", "4,10,2,3,2,0", "2,-1,3,4,2,0", "", "", "", "",
		};
		UISkirmishPresenterClass presenter = Restore(4, watching);
		Check(presenter.State.Watching() && !presenter.State.Is_Playing(0) && presenter.State.Is_Playing(1), "a person who picks Spectator does not play");
		Check(presenter.State.Slots[0].Start == 0 && presenter.State.Slots[0].Team == 0 && !presenter.State.Slots[0].Playing,
			"a spectator keeps no start or team");
		Check(presenter.State.Slots[0].ColorName == "Spectator" && presenter.State.Slots[0].Swatch.empty(), "a spectator's row shows no colour");
		Check(UI_Skirmish_Slot_Text(presenter.State, 0) == "0,-1,0,0,0,0,0,-1", "a spectator is not remembered for the next lobby");
		unsigned int const free_color = Player_Color_From_RGB(RGBClass(10, 200, 90));
		presenter.State.Slots[0].Custom = free_color;
		presenter.State.Slots[1].Custom = free_color;
		presenter.Execute(UIIntent{"pickopen", 1, ""});
		presenter.Execute(UIIntent{"pickok", 0, ""});
		Check(!presenter.State.Picker.Open && presenter.State.Slots[1].Custom != 0, "the hidden color of a spectator bars nobody from a color");
		presenter.Execute(UIIntent{"ok", 0, ""});
		Check(presenter.Choice == UI_SKIRMISH_START && presenter.State.Notice.empty(), "three computers on two teams can start with a spectator");

		char const * const lone[UI_SKIRMISH_MAX_SLOTS] = {"0,-1000,0,0,0,0", "3,11,1,2,1,0", "", "", "", "", "", ""};
		UISkirmishPresenterClass one = Restore(4, lone);
		one.Execute(UIIntent{"ok", 0, ""});
		Check(one.Choice != UI_SKIRMISH_START && one.State.Notice.find("only one") != std::string::npos, "one computer player is not a match to watch");

		char const * const allied[UI_SKIRMISH_MAX_SLOTS] = {"0,-1000,0,0,0,0", "3,11,1,2,1,0", "4,10,2,3,1,0", "", "", "", "", ""};
		UISkirmishPresenterClass team = Restore(4, allied);
		team.Execute(UIIntent{"ok", 0, ""});
		Check(team.Choice != UI_SKIRMISH_START, "computer players on one team are one side");
	}

	// What a mode of the game's own fixes cannot be changed: Team Alliance leaves no row without a team, Unholy Alliance the bases on.
	{
		UISkirmishPresenterClass presenter = Restore(4, FOUR_PLAYERS);
		presenter.State.Teams[0].Disabled = true;
		presenter.State.Slots[0].Team = 1;
		presenter.Execute(UIIntent{"slotteam", 0, "0"});
		Check(presenter.State.Slots[0].Team == 1, "a team the mode bars is refused");
		presenter.Execute(UIIntent{"slotteam", 0, "2"});
		Check(presenter.State.Slots[0].Team == 2, "another team is taken");

		presenter.State.Bases = true;
		presenter.State.Layout.ForceBases = true;
		presenter.Execute(UIIntent{"bases", 0, ""});
		Check(presenter.State.Bases, "a mode played with bases keeps the switch");
		presenter.State.Layout.ForceBases = false;
		presenter.Execute(UIIntent{"bases", 0, ""});
		Check(!presenter.State.Bases, "the bases switch works in another mode");
	}

	// A pin stands on the centre of its start cell, so the pins of two starts that mirror each other mirror each other too.
	{
		UIMapPinSpot const left = UI_Map_Pin_Spot(1, 60, 90, 100, 2, 4, 96, 92);
		UIMapPinSpot const right = UI_Map_Pin_Spot(2, 90, 60, 100, 2, 4, 96, 92);
		Check(std::fabs(left.X - 33.0f / 96.0f) < 0.0001f, "a pin stands on the centre of its cell across");
		Check(std::fabs(left.Y - 21.0f / 92.0f) < 0.0001f, "a pin stands on the centre of its cell down");
		Check(std::fabs(left.X + right.X - 1.0f) < 0.0001f && left.Y == right.Y, "mirrored starts have mirrored pins");
	}

	std::printf("skirmishsetup: %d checks, %d failures\n", Checked, Failures);
	return(Failures == 0 ? 0 : 1);
}
