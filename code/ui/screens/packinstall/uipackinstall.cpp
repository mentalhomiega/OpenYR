/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/packinstall/uipackinstall.h"

#include "strutil.h"

#include <algorithm>


// The bytes in GB or MB with one place, "2.1 GB".
static std::string Size_Text(std::uint64_t bytes)
{
	std::uint64_t const mb = 1024 * 1024;
	bool const large = bytes >= 1000 * mb;
	std::uint64_t const tenths = bytes * 10 / (large ? 1024 * mb : mb);
	return(std::to_string(tenths / 10) + "." + std::to_string(tenths % 10) + (large ? " GB" : " MB"));
}


UIPackInstallPresenterClass::UIPackInstallPresenterClass(UIPackInstallServiceClass & service, std::string const & path, bool or_mod) :
	Service(service),
	OrMod(or_mod)
{
	State.Title = "Add pack";
	State.Text = "Looking into the file...";
	State.Working = true;
	State.Buttons = {UIPackChoice{0, "Stop", false}};
	if (!Service.Look_Begin(path)) {
		Fail("Another mod is being installed. Add the pack when it is done.");
	}
}


void UIPackInstallPresenterClass::Ask(StepType step, std::string const & title, std::string const & text, std::vector<std::string> const & buttons)
{
	Step = step;
	State.Title = title;
	State.Text = text;
	State.Working = false;
	State.Games.clear();
	State.Buttons.clear();
	for (int index = 0; index < (int)buttons.size(); index++) {
		State.Buttons.push_back(UIPackChoice{index, buttons[index], index == 0});
	}
}


void UIPackInstallPresenterClass::Fail(std::string const & text)
{
	Ask(FAILED, "Not added", text, {"OK"});
}


/// <summary>
/// Settles which game the pack goes on: the one it names or its files fit, else the only one there is, else the running one
/// when its rules have every object on the pack's maps. The player is asked when none of these tells.
/// </summary>
void UIPackInstallPresenterClass::Settle_Game(void)
{
	if (Look.Named || Look.Games.size() == 1) {
		Use_Game(Look.Games.front());
		return;
	}

	Offered.clear();
	for (PackGameChoiceType const & game : Look.Games.empty() ? Look.Known : Look.Games) {
		if (game.Installed) {
			Offered.push_back(game);
		}
	}
	if (Offered.empty() && !Look.Games.empty()) {
		Offered = Look.Games;
	}
	std::string const running = Service.Running_Game();
	auto const runs = std::find_if(Offered.begin(), Offered.end(), [&running](PackGameChoiceType const & game) { return(Equals_No_Case(game.Folder, running)); });
	if (Offered.size() == 1) {
		Use_Game(Offered.front());
	} else if (Look.FitsRunning && runs != Offered.end()) {
		Use_Game(*runs);
	} else {
		Ask(WHICH_GAME, "Which game?", "The files do not say which game " + Look.Name + " is for.", {"Cancel"});
		State.Buttons.front().Primary = false;
		for (int index = 0; index < (int)Offered.size(); index++) {
			State.Games.push_back(UIChoice{index, Offered[index].Name});
		}
	}
}


void UIPackInstallPresenterClass::Use_Game(PackGameChoiceType const & game)
{
	// A pack that names its game keeps what its own mod.ini says.
	if (!Look.Named) {
		Service.Choose_Game(game.Folder);
	}
	Game = game;
	ForRunning = Equals_No_Case(game.Folder, Service.Running_Game());
	if (!game.Installed) {
		Ask(GAME_MISSING, game.Name + " is missing", Look.Name + " is for " + game.Name + ", which is not installed. The missions show up once it is installed and on.", {"Add anyway", "Cancel"});
		return;
	}
	Settle_Name();
}


void UIPackInstallPresenterClass::Settle_Name(void)
{
	if (Look.Exists) {
		Ask(EXISTS, "Already installed", Look.Name + " is installed. Update replaces its files.", {"Update", "Keep both", "Cancel"});
		return;
	}
	Settle_Space();
}


void UIPackInstallPresenterClass::Settle_Space(void)
{
	std::string disk;
	std::uint64_t const room = Service.Free_Space(disk);
	if (room != 0 && room < Look.Bytes + Look.Bytes / 50) {
		Ask(NO_SPACE, "Too little space", Look.Name + " needs " + Size_Text(Look.Bytes) + ". Drive " + disk + " has " + Size_Text(room) + " free.", {"Try again", "Cancel"});
		return;
	}
	if (!Service.Unpack_Begin()) {
		Fail("Another mod is being installed. Add the pack when it is done.");
		return;
	}
	Ask(UNPACKING, "Add pack", "Unpacking " + Look.Name + "...", {"Stop"});
	State.Buttons.front().Primary = false;
	State.Working = true;
	State.Percent = 0;
}


void UIPackInstallPresenterClass::Finish(ModInstallResultType const & result)
{
	if (result.Result == ModInstallResultType::CANCELLED) {
		Result = UI_RESULT_CANCELLED;
		return;
	}
	if (result.Result == ModInstallResultType::FAILED) {
		Fail(result.Error);
		return;
	}
	Installed = true;
	Folder = result.Folder;
	Name = result.Name;
	LeftOut = Look.LeftOut;
	if (!ForRunning && Game.Installed) {
		Ask(OTHER_GAME, "Pack added", Name + " is for " + Game.Name + ", which is not on. Start it now to play the missions.", {"Restart now", "Later"});
		return;
	}
	Result = UI_RESULT_ACCEPTED;
}


void UIPackInstallPresenterClass::Execute(UIIntent const & intent)
{
	int choice = -1;
	if (intent.Name == "button") {
		choice = intent.Value;
	} else if (intent.Name == "cancel") {
		// Escape is the last button: Stop, Cancel, Later or OK.
		choice = State.Buttons.empty() ? -1 : State.Buttons.back().Value;
	} else if (intent.Name == "ok") {
		auto const primary = std::find_if(State.Buttons.begin(), State.Buttons.end(), [](UIPackChoice const & each) { return(each.Primary); });
		choice = primary != State.Buttons.end() ? primary->Value : -1;
	} else if (intent.Name == "game") {
		if (Step == WHICH_GAME && intent.Value >= 0 && intent.Value < (int)Offered.size()) {
			PackGameChoiceType const game = Offered[intent.Value];
			Use_Game(game);
		}
		return;
	}
	if (choice < 0) {
		return;
	}

	bool const last = !State.Buttons.empty() && choice == State.Buttons.back().Value;
	switch (Step) {
		case UNPACKING:
			// The result of the stopped install closes the window.
			State.Text = "Stopping...";
			Service.Cancel();
			break;
		case GAME_MISSING:
			last ? (void)(Result = UI_RESULT_CANCELLED) : Settle_Name();
			break;
		case EXISTS:
			if (last) {
				Result = UI_RESULT_CANCELLED;
				break;
			}
			if (choice == 1) {
				Look.Name = Service.Keep_Both();
			}
			Settle_Space();
			break;
		case NO_SPACE:
			last ? (void)(Result = UI_RESULT_CANCELLED) : Settle_Space();
			break;
		case OTHER_GAME:
			Restart = !last;
			Result = UI_RESULT_ACCEPTED;
			break;
		default:
			Result = UI_RESULT_CANCELLED;
			break;
	}
}


void UIPackInstallPresenterClass::Refresh(void)
{
	if (Step == LOOKING && Service.Look_Take(Look)) {
		if (!Look.Error.empty() && OrMod) {
			NoPack = true;
			Result = UI_RESULT_CANCELLED;
		} else if (!Look.Error.empty()) {
			Fail(Look.Error);
		} else {
			Settle_Game();
		}
		return;
	}
	if (Step != UNPACKING) {
		return;
	}
	ModInstallResultType result;
	if (Service.Take_Result(result)) {
		Finish(result);
		return;
	}
	ModInstallStateType const install = Service.Install_State();
	State.Percent = std::max(0, install.Percent);
}
